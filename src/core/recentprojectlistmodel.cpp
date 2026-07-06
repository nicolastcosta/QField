/***************************************************************************
  recentprojectlistmodel.h

 ---------------------
 begin                : 02.1.2020
 copyright            : (C) 2020 by Mathieu Pellerin
 email                : nirvn dot asia at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qfield.h"
#include "qfieldcloudutils.h"
#include "recentprojectlistmodel.h"

#include <QDir>
#include <QSettings>

RecentProjectListModel::RecentProjectListModel( QObject *parent )
  : QAbstractListModel( parent )
{
  reloadModel();
}

QHash<int, QByteArray> RecentProjectListModel::roleNames() const
{
  QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
  roles[ProjectTypeRole] = "ProjectType";
  roles[ProjectTitleRole] = "ProjectTitle";
  roles[ProjectPathRole] = "ProjectPath";
  roles[ProjectThumbnailRole] = "ProjectThumbnail";

  return roles;
}

void RecentProjectListModel::reloadModel()
{
  beginResetModel();
  mRecentProjects.clear();

  QList<RecentProject> projects = recentProjects();
  bool sampleProjectsRemoved = false;
  for ( int i = projects.count() - 1; i >= 0; --i )
  {
    const QString path = projects.at( i ).path;
    if ( path.startsWith( QLatin1String( "http://qfield.org/sample-projects/" ), Qt::CaseInsensitive )
         || path.startsWith( QLatin1String( "https://qfield.org/sample-projects/" ), Qt::CaseInsensitive ) )
    {
      projects.removeAt( i );
      sampleProjectsRemoved = true;
    }
  }

  if ( sampleProjectsRemoved )
    saveRecentProjects( projects );

  const QList<RecentProject> availableProjects = recentProjects( true );
  for ( const RecentProject &project : availableProjects )
  {
    if ( mShowCloudProjects || project.type != CloudProject )
    {
      mRecentProjects.append( project );
    }
  }

  endResetModel();
}

int RecentProjectListModel::rowCount( const QModelIndex &parent ) const
{
  return !parent.isValid() ? static_cast<int>( mRecentProjects.size() ) : 0;
}

QVariant RecentProjectListModel::data( const QModelIndex &index, int role ) const
{
  if ( index.row() >= mRecentProjects.size() || index.row() < 0 )
    return QVariant();

  switch ( static_cast<Role>( role ) )
  {
    case ProjectTypeRole:
      return mRecentProjects.at( index.row() ).type;
    case ProjectTitleRole:
      return mRecentProjects.at( index.row() ).title;
    case ProjectPathRole:
      return mRecentProjects.at( index.row() ).path;
    case ProjectThumbnailRole:
      return mRecentProjects.at( index.row() ).thumbnail;
  }

  return QVariant();
}

void RecentProjectListModel::removeRecentProject( const QString &path )
{
  QList<RecentProject> projects = recentProjects();
  bool removed = false;
  for ( int idx = 0; idx < projects.count(); idx++ )
  {
    if ( projects.at( idx ).path == path )
    {
      projects.removeAt( idx );
      removed = true;
      break;
    }
  }
  if ( removed )
  {
    saveRecentProjects( projects );
  }
}

bool RecentProjectListModel::showCloudProjects() const
{
  return mShowCloudProjects;
}

void RecentProjectListModel::setShowCloudProjects( bool showCloudProjects )
{
  if ( mShowCloudProjects == showCloudProjects )
    return;

  mShowCloudProjects = showCloudProjects;
  emit showCloudProjectsChanged();
  reloadModel();
}

QList<RecentProjectListModel::RecentProject> RecentProjectListModel::recentProjects( bool skipNonAvailable )
{
  QList<RecentProject> projects;

  QSettings settings;
  const QString qfieldCloudUsername = QSettings().value( QStringLiteral( "/QFieldCloud/username" ) ).toString();
  const QString qdieldCloudLocalDirectory = QFieldCloudUtils::localCloudDirectory();

  settings.beginGroup( "/qgis/recentProjects" );

  const QStringList projectKeysList = settings.childGroups();
  QList<int> projectKeys;
  // This is overdoing it since we're clipping the recent projects list to five items at the moment, but might as well be futureproof
  for ( const QString &key : projectKeysList )
  {
    projectKeys.append( key.toInt() );
  }
  for ( int i = 0; i < projectKeys.count(); i++ )
  {
    settings.beginGroup( QString::number( projectKeys.at( i ) ) );

    const QString path = settings.value( QStringLiteral( "path" ) ).toString();
    const QFileInfo fi( path );

    bool skip = false;
    ProjectType type = LocalDataset;
    if ( path.startsWith( qdieldCloudLocalDirectory ) )
    {
      if ( skipNonAvailable && ( !fi.exists() || !path.startsWith( QStringLiteral( "%1%2%3%2" ).arg( qdieldCloudLocalDirectory, QDir::separator(), qfieldCloudUsername ) ) ) )
      {
        skip = true;
      }

      type = CloudProject;
    }
    else if ( path.startsWith( "http://", Qt::CaseInsensitive ) || path.startsWith( "https://", Qt::CaseInsensitive ) )
    {
      type = LinkProject;
    }
    else if ( SUPPORTED_PROJECT_EXTENSIONS.contains( fi.suffix() ) )
    {
      if ( skipNonAvailable && !fi.exists() )
      {
        skip = true;
      }

      type = LocalProject;
    }
    else
    {
      if ( skipNonAvailable && !fi.exists() )
      {
        skip = true;
      }

      type = LocalDataset;
    }

    if ( !skip )
    {
      projects.append( RecentProject( type,
                                      settings.value( QStringLiteral( "title" ) ).toString(),
                                      path,
                                      settings.value( QStringLiteral( "thumbnail" ) ).toString() ) );
    }

    settings.endGroup();
  }
  settings.endGroup();

  return projects;
}

void RecentProjectListModel::saveRecentProjects( const QList<RecentProject> &projects )
{
  QSettings settings;
  settings.remove( QStringLiteral( "/qgis/recentProjects" ) );
  for ( int idx = 0; idx < projects.count() && idx < 5; idx++ )
  {
    settings.beginGroup( QStringLiteral( "/qgis/recentProjects/%1" ).arg( idx ) );
    settings.setValue( QStringLiteral( "title" ), projects.at( idx ).title );
    settings.setValue( QStringLiteral( "path" ), projects.at( idx ).path );
    settings.setValue( QStringLiteral( "thumbnail" ), projects.at( idx ).thumbnail );
    settings.endGroup();
  }
}
